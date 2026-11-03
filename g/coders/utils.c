/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: jcamarer <jcamarer@student.42urduliz.co    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/09/09 16:36:45 by jcamarer          #+#    #+#             */
/*   Updated: 2026/09/15 13:01:26 by jcamarer         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

long	get_time(void)
{
	struct timeval	tv;

	gettimeofday(&tv, NULL);
	return ((tv.tv_sec * 1000) + (tv.tv_usec / 1000));
}

int	check_stop(t_coder *coder)
{
	int	status;

	pthread_mutex_lock(coder->stop_mutex);
	status = *(coder->stop_flag);
	pthread_mutex_unlock(coder->stop_mutex);
	return (status);
}

int	check_compiles(t_coder *coder)
{
	int	count;

	pthread_mutex_lock(&coder->mutex);
	count = coder->compile_counter;
	pthread_mutex_unlock(&coder->mutex);
	return (count);
}

long	get_last_compile(t_coder *coder)
{
	long	time;

	pthread_mutex_lock(&coder->mutex);
	time = coder->last_compile_start;
	pthread_mutex_unlock(&coder->mutex);
	return (time);
}

void	ft_usleep(long time_in_ms)
{
	long	start;

	start = get_time();
	while ((get_time() - start) < time_in_ms)
		usleep(500);
}
